// Part of the APK.audio project — http://APK.audio — made by Anthony Kuzub
// MIT Licence. Full text in LICENSE at the root.
//
// The page's beskarHmacHex / canonicalUri (src/webpage.cpp) must agree with
// lib/beskar_core/src/hmac_sha256.h + api_auth.h, or every control is a 401.
// Pulls the functions out of the raw literal and checks them against the
// RFC 4231 #2, a key longer than a block (vs. python3 hmac) and the
// vector test/test_auth uses.   node tools/check_page_hmac.mjs
import { readFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { dirname, join } from 'node:path';

const here = dirname(fileURLToPath(import.meta.url));
const src = readFileSync(join(here, '..', 'src', 'webpage.cpp'), 'utf8');
const start = src.indexOf('function beskarSha256(');
const end = src.indexOf('async function control(');
if (start < 0 || end < 0) { console.error('✗ beskarSha256 / control() not found in src/webpage.cpp'); process.exit(1); }
const location = { href: 'http://192.0.2.1/' };
const { beskarHmacHex, canonicalUri } = new Function('location',
  src.slice(start, end) + '; return { beskarHmacHex, canonicalUri };')(location);

const cases = [
  ['RFC 4231 #2', beskarHmacHex('Jefe', 'what do ya want for nothing?'),
   '5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843'],
  ['key longer than a block', beskarHmacHex('k'.repeat(100), 'Test Using Larger Than Block-Size Key'),
   'a5d81dde3923c7c8898faecb702b7ae392a13d0a88a45cc5a3bb4da80f466b88'],
  ['test_auth vector', beskarHmacHex('bench-secret',
     '00112233445566778899aabbccddeeff\n' + canonicalUri('/set_param?type=bldc_speed&value=150')),
   '1133fe5f43752b0b4099a1464fcfefd1a09684849a29d5c5ae4da90af4448cdb'],
  ['canonical uri, no query', canonicalUri('/emergency_stop'), '/emergency_stop'],
  ['canonical uri, decoded', canonicalUri('/action?name=a%20b&x=1'), '/action?name=a b&x=1'],
];
let failed = 0;
for (const [name, got, want] of cases) {
  const ok = got === want;
  if (!ok) failed++;
  console.log(`${ok ? '✓' : '✗'} ${name}${ok ? '' : `: ${got} ≠ ${want}`}`);
}
process.exit(failed ? 1 : 0);
