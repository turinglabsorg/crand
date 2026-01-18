/**
 * True Random Number Generator
 * 
 * This program generates true random numbers using Linux's /dev/urandom device,
 * which provides cryptographically secure random numbers from the kernel's entropy pool.
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>

#define DEFAULT_COUNT 10
#define RANDOM_DEVICE "/dev/urandom"

/**
 * Read true random bytes from /dev/urandom
 * 
 * @param buffer Pointer to buffer to fill with random bytes
 * @param size Number of bytes to read
 * @return 0 on success, -1 on failure
 */
int get_random_bytes(void *buffer, size_t size) {
    FILE *fp = fopen(RANDOM_DEVICE, "rb");
    if (fp == NULL) {
        fprintf(stderr, "Error: Cannot open %s: %s\n", RANDOM_DEVICE, strerror(errno));
        return -1;
    }

    size_t bytes_read = fread(buffer, 1, size, fp);
    fclose(fp);

    if (bytes_read != size) {
        fprintf(stderr, "Error: Could only read %zu of %zu bytes\n", bytes_read, size);
        return -1;
    }

    return 0;
}

/**
 * Generate a random unsigned 32-bit integer
 * 
 * @param value Pointer to store the random value
 * @return 0 on success, -1 on failure
 */
int random_uint32(uint32_t *value) {
    return get_random_bytes(value, sizeof(uint32_t));
}

/**
 * Generate a random unsigned 64-bit integer
 * 
 * @param value Pointer to store the random value
 * @return 0 on success, -1 on failure
 */
int random_uint64(uint64_t *value) {
    return get_random_bytes(value, sizeof(uint64_t));
}

/**
 * Generate a random integer in range [min, max] (inclusive)
 * 
 * @param min Minimum value (inclusive)
 * @param max Maximum value (inclusive)
 * @param value Pointer to store the random value
 * @return 0 on success, -1 on failure
 */
int random_range(int min, int max, int *value) {
    if (min > max) {
        fprintf(stderr, "Error: min (%d) must be <= max (%d)\n", min, max);
        return -1;
    }

    uint32_t random_value;
    if (random_uint32(&random_value) != 0) {
        return -1;
    }

    uint32_t range = (uint32_t)(max - min + 1);
    *value = min + (int)(random_value % range);
    return 0;
}

/**
 * Generate a random double in range [0.0, 1.0)
 * 
 * @param value Pointer to store the random value
 * @return 0 on success, -1 on failure
 */
int random_double(double *value) {
    uint64_t random_value;
    if (random_uint64(&random_value) != 0) {
        return -1;
    }

    // Convert to double in range [0.0, 1.0)
    *value = (double)random_value / (double)UINT64_MAX;
    return 0;
}

void print_usage(const char *program_name) {
    printf("Usage: %s [OPTIONS]\n\n", program_name);
    printf("Generate true random numbers using /dev/urandom\n\n");
    printf("Options:\n");
    printf("  -c, --count N     Generate N random numbers (default: %d)\n", DEFAULT_COUNT);
    printf("  -r, --range MIN MAX  Generate numbers in range [MIN, MAX]\n");
    printf("  -f, --float       Generate floating-point numbers in [0.0, 1.0)\n");
    printf("  -b, --bytes N     Generate N random bytes (hexadecimal output)\n");
    printf("  -h, --help        Show this help message\n\n");
    printf("Examples:\n");
    printf("  %s                    Generate 10 random 32-bit integers\n", program_name);
    printf("  %s -c 5               Generate 5 random 32-bit integers\n", program_name);
    printf("  %s -c 5 -r 1 100      Generate 5 random numbers between 1 and 100\n", program_name);
    printf("  %s -c 5 -f            Generate 5 random floats between 0.0 and 1.0\n", program_name);
    printf("  %s -b 32              Generate 32 random bytes (for keys, etc.)\n", program_name);
}

int main(int argc, char *argv[]) {
    int count = DEFAULT_COUNT;
    int use_range = 0;
    int range_min = 0, range_max = 0;
    int use_float = 0;
    int byte_count = 0;

    // Parse command line arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "-c") == 0 || strcmp(argv[i], "--count") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: -c requires a number\n");
                return 1;
            }
            count = atoi(argv[++i]);
            if (count <= 0) {
                fprintf(stderr, "Error: Count must be positive\n");
                return 1;
            }
        } else if (strcmp(argv[i], "-r") == 0 || strcmp(argv[i], "--range") == 0) {
            if (i + 2 >= argc) {
                fprintf(stderr, "Error: -r requires MIN and MAX values\n");
                return 1;
            }
            range_min = atoi(argv[++i]);
            range_max = atoi(argv[++i]);
            use_range = 1;
        } else if (strcmp(argv[i], "-f") == 0 || strcmp(argv[i], "--float") == 0) {
            use_float = 1;
        } else if (strcmp(argv[i], "-b") == 0 || strcmp(argv[i], "--bytes") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: -b requires a number\n");
                return 1;
            }
            byte_count = atoi(argv[++i]);
            if (byte_count <= 0) {
                fprintf(stderr, "Error: Byte count must be positive\n");
                return 1;
            }
        } else {
            fprintf(stderr, "Error: Unknown option '%s'\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }

    // Generate random bytes mode
    if (byte_count > 0) {
        unsigned char *buffer = malloc(byte_count);
        if (buffer == NULL) {
            fprintf(stderr, "Error: Memory allocation failed\n");
            return 1;
        }

        if (get_random_bytes(buffer, byte_count) != 0) {
            free(buffer);
            return 1;
        }

        printf("Random bytes (%d):\n", byte_count);
        for (int i = 0; i < byte_count; i++) {
            printf("%02x", buffer[i]);
            if ((i + 1) % 32 == 0) printf("\n");
        }
        if (byte_count % 32 != 0) printf("\n");

        free(buffer);
        return 0;
    }

    // Generate random numbers
    printf("Generating %d true random number%s:\n\n", count, count > 1 ? "s" : "");

    for (int i = 0; i < count; i++) {
        if (use_float) {
            double value;
            if (random_double(&value) != 0) {
                return 1;
            }
            printf("[%d] %.15f\n", i + 1, value);
        } else if (use_range) {
            int value;
            if (random_range(range_min, range_max, &value) != 0) {
                return 1;
            }
            printf("[%d] %d\n", i + 1, value);
        } else {
            uint32_t value;
            if (random_uint32(&value) != 0) {
                return 1;
            }
            printf("[%d] %u\n", i + 1, value);
        }
    }

    return 0;
}
