#ifndef PASSWORD_UTILS_H
#define PASSWORD_UTILS_H

#include <sodium.h>

/*
 * password_utils — thin wrapper around libsodium's Argon2id pwhash,
 * mirroring the Java BCrypt-based PasswordUtils class.
 *
 * Requires: libsodium (apt install libsodium-dev)
 * Link with: -lsodium
 *
 * Hash format stored in the DB / JSON is the libsodium ASCII string
 * (looks like "$argon2id$v=19$..."), similar to a BCrypt "$2a$..." string.
 * It is self-describing, so verify() never needs to know the parameters.
 *
 * BCRYPT_ROUNDS analogue:
 *   OPSLIMIT and MEMLIMIT below control the work factor.
 *   crypto_pwhash_OPSLIMIT_SENSITIVE / MEMLIMIT_SENSITIVE ≈ BCrypt rounds=12.
 *   Increase to *_INTERACTIVE for login flows, *_SENSITIVE for high-value data.
 */

 
#define PW_OPSLIMIT  crypto_pwhash_OPSLIMIT_SENSITIVE
#define PW_MEMLIMIT  crypto_pwhash_MEMLIMIT_SENSITIVE
#define PW_ALG       crypto_pwhash_ALG_ARGON2ID13

 
int password_utils_init(void);

 
int password_hash(const char *plain, char *out, size_t out_len);

/*
 * password_verify — verify a plain-text password against a stored hash.
 *
 *   plain   — null-terminated input password
 *   hashed  — the ASCII hash string produced by password_hash()
 *
 * Returns  1 if the password matches (true),
 *          0 if it does not match or either argument is NULL.
 *
 * Mirrors: PasswordUtils.verify(String plainPassword, String hashedPassword)
 */
int password_verify(const char *plain, const char *hashed);

#endif  
 
int password_is_bcrypt(const char *hashed);
int password_verify_bcrypt(const char *plain, const char *hashed);
