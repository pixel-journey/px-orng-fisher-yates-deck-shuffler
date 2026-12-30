import assert from "node:assert/strict";
import test from "node:test";
import { U32_MAX, rollFromUint32, shuffle } from "./shuffle.ts";

test("modulus 2 keeps the last uint32, and 16 rejects stop the shuffle", () => {
  assert.equal(rollFromUint32(U32_MAX, 2), 1);
  assert.equal(rollFromUint32(U32_MAX, 52), "reject");
  assert.throws(() => rollFromUint32(U32_MAX, 1), /bad modulus/);
  assert.throws(() => rollFromUint32(U32_MAX, 53), /bad modulus/);

  let calls = 0;
  assert.throws(
    () =>
      shuffle("00".repeat(32), () => {
        calls += 1;
        return "ff".repeat(32);
      }),
    /reject cap/,
  );
  assert.equal(calls, 16);
});
