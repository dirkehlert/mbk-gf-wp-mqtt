#!/usr/bin/env python3
"""Compile the real token encoder; verify independently with OpenSSL Ed25519.

Requires a C/C++ compiler and OpenSSL 3. No network or device credentials used.
"""
import base64
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class MqttAuthTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory(prefix="meshcore-mqtt-auth-")
        cls.work = Path(cls.tmp.name)
        cls.binary = cls.work / "auth"
        cls.openssl = shutil.which("openssl")
        if not cls.openssl:
            raise RuntimeError("OpenSSL 3 is required")
        objects = []
        for source in ("keypair", "sign", "verify", "sha512", "ge", "sc", "fe"):
            obj = cls.work / (source + ".o")
            subprocess.run(["cc", "-O2", "-c", str(ROOT / "lib/ed25519" / (source + ".c")),
                            "-o", str(obj)], check=True)
            objects.append(str(obj))
        subprocess.run(["c++", "-std=c++11", "-I", str(ROOT / "src"),
                        "-I", str(ROOT / "lib/ed25519"), str(ROOT / "tools/testdata/mqtt_auth_fixture.cpp"),
                        *objects, "-o", str(cls.binary)], check=True)
        # PKCS#8 DER for an independent standard Ed25519 seed (00..1f).
        cls.key = cls.work / "test-key.der"
        cls.key.write_bytes(bytes.fromhex("302e020100300506032b657004220420") + bytes(range(32)))

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def token(self, host="collector1.dutchmeshcore.nl", now=1793556000, capacity=640):
        return subprocess.run([str(self.binary), host, str(now), str(capacity)],
                              capture_output=True, text=True)

    def test_claims_and_independent_signature(self):
        for host in ("collector1.dutchmeshcore.nl", "collector2.dutchmeshcore.nl"):
            with self.subTest(host=host):
                result = self.token(host)
                self.assertEqual(result.returncode, 0)
                header, payload, signature = result.stdout.strip().split(".")
                decode = lambda s: json.loads(base64.urlsafe_b64decode(s + "=" * (-len(s) % 4)))
                self.assertEqual(decode(header), {"alg": "Ed25519", "typ": "JWT"})
                claims = decode(payload)
                self.assertEqual(claims["aud"], host)
                self.assertEqual(claims["iat"], 1793556000)
                self.assertEqual(claims["exp"], 1793559600)
                public = subprocess.check_output([self.openssl, "pkey", "-inform", "DER", "-in",
                                                  str(self.key), "-pubout", "-outform", "DER"])[-32:]
                self.assertEqual(claims["publicKey"], public.hex().upper())
                message = self.work / "message"
                message.write_bytes(f"{header}.{payload}".encode())
                expected = subprocess.check_output([self.openssl, "pkeyutl", "-sign", "-rawin",
                                                    "-inkey", str(self.key), "-keyform", "DER",
                                                    "-in", str(message)])
                self.assertEqual(signature, expected.hex().upper())
                self.assertNotIn("=", header + payload)

    def test_rejects_invalid_time_and_json_injection(self):
        for now in (0, 1699999999, 4294967295):
            self.assertEqual(self.token(now=now).returncode, 1)
        for host in ("", 'broker\",\"evil\":true', "a" * 128, "https://broker"):
            self.assertEqual(self.token(host=host).returncode, 1)

    def test_buffer_boundaries(self):
        token = self.token().stdout.strip()
        self.assertEqual(self.token(capacity=len(token)).returncode, 1)
        self.assertEqual(self.token(capacity=len(token) + 1).returncode, 0)
        for capacity in (0, 1, 64, 128):
            self.assertEqual(self.token(capacity=capacity).returncode, 1)


if __name__ == "__main__":
    unittest.main()
