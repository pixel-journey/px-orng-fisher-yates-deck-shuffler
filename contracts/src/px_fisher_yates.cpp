#include <eosio/action.hpp>
#include <eosio/crypto.hpp>
#include <eosio/eosio.hpp>
#include <algorithm>
#include <array>
#include <string>
#include <tuple>
#include <vector>

using namespace eosio;

/**
 * Educational 52-card Fisher-Yates deck shuffler using an orng.wax VRF root seed.
 *
 * Teaches:
 * - Obtaining the root seed strictly from orng.wax VRF (requestrand -> receiverand / randnotify)
 * - Expanding the VRF root seed via chained eosio::sha256(prev_seed || step_le4) into sub-seeds
 * - Unbiased Fisher-Yates shuffle with rejection sampling (no modulo bias) and bounded MAX_REJECTS
 * - RAM hygiene via clearjob()
 *
 * Educational example — not deployed on mainnet and not audited.
 */
CONTRACT px_fisher_yates : public contract {
public:
    using contract::contract;

    static constexpr name ORNG_CONTRACT = "orng.wax"_n;
    static constexpr uint32_t DECK_SIZE = 52;
    static constexpr uint32_t MAX_REJECTS = 32;

    struct [[eosio::table]] deck_job {
        uint64_t assoc_id = 0;
        name player;
        bool resolved = false;
        std::vector<uint8_t> deck; // 52 shuffled card IDs (0..51)

        uint64_t primary_key() const { return assoc_id; }
    };

    using jobs_table = multi_index<"deckjobs"_n, deck_job>;

    [[eosio::action]]
    void requestdeck(uint64_t assoc_id, const name& player, uint64_t signing_value) {
        require_auth(player);
        check(signing_value > 0, "signing_value must be non-zero");

        jobs_table jobs(get_self(), get_self().value);
        check(jobs.find(assoc_id) == jobs.end(), "assoc_id already exists");

        jobs.emplace(player, [&](auto& j) {
            j.assoc_id = assoc_id;
            j.player = player;
            j.resolved = false;
        });

        action(
            permission_level{get_self(), "active"_n},
            ORNG_CONTRACT,
            "requestrand"_n,
            std::make_tuple(assoc_id, signing_value, get_self())
        ).send();
    }

    [[eosio::action]]
    void receiverand(uint64_t assoc_id, const checksum256& random_value) {
        require_auth(ORNG_CONTRACT);
        resolve_shuffle(assoc_id, random_value);
    }

    [[eosio::on_notify("orng.wax::randnotify")]]
    void on_randnotify(const name& dapp, uint64_t assoc_id, const checksum256& random_value) {
        check(get_first_receiver() == ORNG_CONTRACT, "unexpected oracle contract");
        if (dapp != get_self()) return;
        resolve_shuffle(assoc_id, random_value);
    }

    [[eosio::action]]
    void clearjob(uint64_t assoc_id) {
        jobs_table jobs(get_self(), get_self().value);
        auto it = jobs.find(assoc_id);
        check(it != jobs.end() && it->resolved, "resolved job not found");
        check(has_auth(it->player) || has_auth(get_self()), "missing authority");
        jobs.erase(it);
    }

private:
    static uint32_t read_le32(const std::array<uint8_t, 32>& b, size_t off) {
        return static_cast<uint32_t>(b[off]) |
               (static_cast<uint32_t>(b[off + 1]) << 8) |
               (static_cast<uint32_t>(b[off + 2]) << 16) |
               (static_cast<uint32_t>(b[off + 3]) << 24);
    }

    static checksum256 next_seed(const checksum256& prev, uint32_t counter) {
        const auto bytes = prev.extract_as_byte_array();
        char buf[36];
        for (size_t i = 0; i < 32; ++i) buf[i] = static_cast<char>(bytes[i]);
        buf[32] = static_cast<char>(counter & 0xFFU);
        buf[33] = static_cast<char>((counter >> 8) & 0xFFU);
        buf[34] = static_cast<char>((counter >> 16) & 0xFFU);
        buf[35] = static_cast<char>((counter >> 24) & 0xFFU);
        return sha256(buf, sizeof(buf));
    }

    void resolve_shuffle(uint64_t assoc_id, const checksum256& vrf_root) {
        jobs_table jobs(get_self(), get_self().value);
        auto it = jobs.find(assoc_id);
        check(it != jobs.end() && !it->resolved, "unresolved job not found");

        std::vector<uint8_t> deck(DECK_SIZE);
        for (uint32_t i = 0; i < DECK_SIZE; ++i) {
            deck[i] = static_cast<uint8_t>(i);
        }

        checksum256 stream = vrf_root;
        uint32_t counter = 0;
        size_t offset = 0;
        uint32_t total_rejects = 0;

        for (uint32_t i = DECK_SIZE - 1; i > 0; --i) {
            const uint32_t bound = i + 1U;
            const uint32_t threshold = (UINT32_MAX - bound + 1U) % bound;

            uint32_t chosen = 0;
            while (true) {
                if (offset >= 32) {
                    stream = next_seed(stream, ++counter);
                    offset = 0;
                }
                const auto bytes = stream.extract_as_byte_array();
                const uint32_t cand = read_le32(bytes, offset);
                offset += 4;
                if (cand >= threshold) {
                    chosen = cand % bound;
                    break;
                }
                ++total_rejects;
                check(total_rejects <= MAX_REJECTS, "rejection sampling cap exceeded");
            }
            std::swap(deck[i], deck[chosen]);
        }

        jobs.modify(it, same_payer, [&](auto& j) {
            j.resolved = true;
            j.deck = deck;
        });
    }
};
