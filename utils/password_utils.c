#include "password_utils.h"
#include <stdio.h>
#include <string.h>

/* ── Init ────────────────────────────────────────────────────────────────── */

int password_utils_init(void) {
    if (sodium_init() < 0) {
        fprintf(stderr, "[PasswordUtils] sodium_init() failed — libsodium unavailable\n");
        return -1;
    }
    return 0;
}

/* ── Hash ────────────────────────────────────────────────────────────────── */

/*
 * Mirrors: PasswordUtils.hash(String plainPassword)
 *
 *   - Throws IllegalArgumentException for blank input → I return -1
 *   - Returns BCrypt hash string                      → I fill `out`
 */
int password_hash(const char *plain, char *out, size_t out_len) {
    
    if (!plain || plain[0] == '\0') {
        fprintf(stderr, "[PasswordUtils] Password must not be blank\n");
        return -1;
    }

   
    const char *p = plain;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    if (*p == '\0') {
        fprintf(stderr, "[PasswordUtils] Password must not be blank (whitespace only)\n");
        return -1;
    }

    
    if (out_len < crypto_pwhash_STRBYTES) {
        fprintf(stderr, "[PasswordUtils] Output buffer too small (need %zu bytes)\n",
                (size_t)crypto_pwhash_STRBYTES);
        return -2;
    }

    
    if (crypto_pwhash_str(out, plain, strlen(plain),
                          PW_OPSLIMIT, PW_MEMLIMIT) != 0) {
        fprintf(stderr, "[PasswordUtils] crypto_pwhash_str failed (out of memory?)\n");
        return -2;
    }

    return 0;
}

/* ── Verify ──────────────────────────────────────────────────────────────── */

 
int password_verify(const char *plain, const char *hashed) {
   
    if (!plain || !hashed) return 0;

    /*
     * crypto_pwhash_str_verify returns:
     *    0  — password matches
     *   -1  — mismatch OR invalid hash string (mirrors the catch block)
     *
     * I intentionally return 0 (false) for both mismatch and bad hash,
     * matching the Java catch(IllegalArgumentException) { return false; }.
     */
    return crypto_pwhash_str_verify(hashed, plain, strlen(plain)) == 0 ? 1 : 0;
}
int password_is_bcrypt(const char *hashed) {
    if (!hashed) return 0;
    return (strncmp(hashed, "$2a$", 4) == 0 ||
            strncmp(hashed, "$2b$", 4) == 0 ||
            strncmp(hashed, "$2y$", 4) == 0);
}

int password_verify_bcrypt(const char *plain, const char *hashed) {
    (void)plain; (void)hashed;
    fprintf(stderr, "[PasswordUtils] BCrypt hash detected. Please re-register.\n");
    return -1;
}
