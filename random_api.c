/**
 * Random Number Generator REST API
 * 
 * A REST API server that provides true random numbers using Linux's /dev/urandom
 * Built with the Ulfius HTTP Framework
 * 
 * Endpoints:
 *   GET /                     - API info
 *   GET /random               - Get random numbers (query params: count, min, max, format)
 *   GET /random/bytes         - Get random bytes (query param: count)
 *   GET /health               - Health check
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <ulfius.h>
#include <jansson.h>

#define DEFAULT_PORT 8080
#define RANDOM_DEVICE "/dev/urandom"
#define DEFAULT_COUNT 10
#define MAX_COUNT 10000
#define MAX_BYTES 1024

// Global instance for signal handling
static struct _u_instance *global_instance = NULL;

/**
 * Read true random bytes from /dev/urandom
 */
int get_random_bytes(void *buffer, size_t size) {
    FILE *fp = fopen(RANDOM_DEVICE, "rb");
    if (fp == NULL) {
        return -1;
    }
    size_t bytes_read = fread(buffer, 1, size, fp);
    fclose(fp);
    return (bytes_read == size) ? 0 : -1;
}

/**
 * Generate a random unsigned 32-bit integer
 */
int random_uint32(uint32_t *value) {
    return get_random_bytes(value, sizeof(uint32_t));
}

/**
 * Generate a random integer in range [min, max] (inclusive)
 */
int random_range(int64_t min, int64_t max, int64_t *value) {
    if (min > max) return -1;
    
    uint32_t random_value;
    if (random_uint32(&random_value) != 0) return -1;
    
    uint64_t range = (uint64_t)(max - min + 1);
    *value = min + (int64_t)(random_value % range);
    return 0;
}

/**
 * Signal handler for graceful shutdown
 */
void signal_handler(int sig) {
    if (global_instance != NULL) {
        printf("\n🛑 Shutting down server...\n");
        ulfius_stop_framework(global_instance);
    }
}

/**
 * GET / - API Information
 */
int callback_root(const struct _u_request *request, struct _u_response *response, void *user_data) {
    json_t *json_body = json_pack("{s:s, s:s, s:s, s:[s,s,s,s]}",
        "name", "Random Number Generator API",
        "version", "1.0.0",
        "description", "Generate true random numbers using /dev/urandom",
        "endpoints",
            "GET /",
            "GET /random?count=N&min=MIN&max=MAX&format=json|text",
            "GET /random/bytes?count=N",
            "GET /health"
    );
    
    ulfius_set_json_body_response(response, 200, json_body);
    json_decref(json_body);
    return U_CALLBACK_CONTINUE;
}

/**
 * GET /health - Health Check
 */
int callback_health(const struct _u_request *request, struct _u_response *response, void *user_data) {
    json_t *json_body = json_pack("{s:s, s:s}",
        "status", "healthy",
        "random_source", RANDOM_DEVICE
    );
    
    ulfius_set_json_body_response(response, 200, json_body);
    json_decref(json_body);
    return U_CALLBACK_CONTINUE;
}

/**
 * GET /random - Generate Random Numbers
 * Query parameters:
 *   count  - Number of random numbers (default: 10, max: 10000)
 *   min    - Minimum value (default: 0)
 *   max    - Maximum value (default: UINT32_MAX)
 *   format - Output format: "json" or "text" (default: json)
 */
int callback_random(const struct _u_request *request, struct _u_response *response, void *user_data) {
    // Parse query parameters
    const char *count_str = u_map_get(request->map_url, "count");
    const char *min_str = u_map_get(request->map_url, "min");
    const char *max_str = u_map_get(request->map_url, "max");
    const char *format_str = u_map_get(request->map_url, "format");
    
    int count = count_str ? atoi(count_str) : DEFAULT_COUNT;
    int64_t min_val = min_str ? atoll(min_str) : 0;
    int64_t max_val = max_str ? atoll(max_str) : UINT32_MAX;
    int use_text = (format_str && strcmp(format_str, "text") == 0);
    
    // Validate parameters
    if (count <= 0 || count > MAX_COUNT) {
        json_t *error = json_pack("{s:s, s:i}",
            "error", "Invalid count parameter (must be 1-10000)",
            "max_allowed", MAX_COUNT
        );
        ulfius_set_json_body_response(response, 400, error);
        json_decref(error);
        return U_CALLBACK_CONTINUE;
    }
    
    if (min_val > max_val) {
        json_t *error = json_pack("{s:s}",
            "error", "min must be less than or equal to max"
        );
        ulfius_set_json_body_response(response, 400, error);
        json_decref(error);
        return U_CALLBACK_CONTINUE;
    }
    
    // Generate random numbers
    json_t *numbers = json_array();
    char *text_output = NULL;
    size_t text_size = 0;
    FILE *text_stream = NULL;
    
    if (use_text) {
        text_stream = open_memstream(&text_output, &text_size);
    }
    
    for (int i = 0; i < count; i++) {
        int64_t value;
        if (random_range(min_val, max_val, &value) != 0) {
            json_decref(numbers);
            if (text_stream) { fclose(text_stream); free(text_output); }
            
            json_t *error = json_pack("{s:s}",
                "error", "Failed to generate random number"
            );
            ulfius_set_json_body_response(response, 500, error);
            json_decref(error);
            return U_CALLBACK_CONTINUE;
        }
        
        if (use_text) {
            fprintf(text_stream, "%ld\n", value);
        } else {
            json_array_append_new(numbers, json_integer(value));
        }
    }
    
    if (use_text) {
        fclose(text_stream);
        ulfius_set_string_body_response(response, 200, text_output);
        u_map_put(response->map_header, "Content-Type", "text/plain");
        free(text_output);
        json_decref(numbers);
    } else {
        json_t *json_body = json_pack("{s:i, s:I, s:I, s:o}",
            "count", count,
            "min", min_val,
            "max", max_val,
            "numbers", numbers
        );
        ulfius_set_json_body_response(response, 200, json_body);
        json_decref(json_body);
    }
    
    return U_CALLBACK_CONTINUE;
}

/**
 * GET /random/bytes - Generate Random Bytes
 * Query parameters:
 *   count - Number of bytes (default: 32, max: 1024)
 */
int callback_random_bytes(const struct _u_request *request, struct _u_response *response, void *user_data) {
    const char *count_str = u_map_get(request->map_url, "count");
    int count = count_str ? atoi(count_str) : 32;
    
    // Validate
    if (count <= 0 || count > MAX_BYTES) {
        json_t *error = json_pack("{s:s, s:i}",
            "error", "Invalid count parameter (must be 1-1024)",
            "max_allowed", MAX_BYTES
        );
        ulfius_set_json_body_response(response, 400, error);
        json_decref(error);
        return U_CALLBACK_CONTINUE;
    }
    
    // Generate random bytes
    unsigned char *buffer = malloc(count);
    if (buffer == NULL || get_random_bytes(buffer, count) != 0) {
        free(buffer);
        json_t *error = json_pack("{s:s}",
            "error", "Failed to generate random bytes"
        );
        ulfius_set_json_body_response(response, 500, error);
        json_decref(error);
        return U_CALLBACK_CONTINUE;
    }
    
    // Convert to hex string
    char *hex = malloc(count * 2 + 1);
    for (int i = 0; i < count; i++) {
        sprintf(hex + i * 2, "%02x", buffer[i]);
    }
    hex[count * 2] = '\0';
    
    json_t *json_body = json_pack("{s:i, s:s}",
        "bytes", count,
        "hex", hex
    );
    
    ulfius_set_json_body_response(response, 200, json_body);
    json_decref(json_body);
    free(buffer);
    free(hex);
    
    return U_CALLBACK_CONTINUE;
}

/**
 * Default 404 handler
 */
int callback_default(const struct _u_request *request, struct _u_response *response, void *user_data) {
    json_t *error = json_pack("{s:s, s:s}",
        "error", "Not Found",
        "path", request->http_url
    );
    ulfius_set_json_body_response(response, 404, error);
    json_decref(error);
    return U_CALLBACK_CONTINUE;
}

void print_usage(const char *program_name) {
    printf("Usage: %s [OPTIONS]\n\n", program_name);
    printf("Random Number Generator REST API Server\n\n");
    printf("Options:\n");
    printf("  -p, --port PORT    Port to listen on (default: %d)\n", DEFAULT_PORT);
    printf("  -h, --help         Show this help message\n\n");
    printf("Endpoints:\n");
    printf("  GET /                          API information\n");
    printf("  GET /random                    Generate random numbers\n");
    printf("      ?count=N                   Number of values (default: 10, max: 10000)\n");
    printf("      &min=MIN                   Minimum value (default: 0)\n");
    printf("      &max=MAX                   Maximum value (default: 4294967295)\n");
    printf("      &format=json|text          Output format (default: json)\n");
    printf("  GET /random/bytes              Generate random bytes\n");
    printf("      ?count=N                   Number of bytes (default: 32, max: 1024)\n");
    printf("  GET /health                    Health check\n");
}

int main(int argc, char *argv[]) {
    int port = DEFAULT_PORT;
    
    // Parse arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "-p") == 0 || strcmp(argv[i], "--port") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: -p requires a port number\n");
                return 1;
            }
            port = atoi(argv[++i]);
            if (port <= 0 || port > 65535) {
                fprintf(stderr, "Error: Invalid port number\n");
                return 1;
            }
        }
    }
    
    struct _u_instance instance;
    
    // Initialize instance
    if (ulfius_init_instance(&instance, port, NULL, NULL) != U_OK) {
        fprintf(stderr, "Error: Failed to initialize ulfius instance\n");
        return 1;
    }
    
    global_instance = &instance;
    
    // Set up signal handlers for graceful shutdown
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    // Register endpoints
    ulfius_add_endpoint_by_val(&instance, "GET", "/", NULL, 0, &callback_root, NULL);
    ulfius_add_endpoint_by_val(&instance, "GET", "/health", NULL, 0, &callback_health, NULL);
    ulfius_add_endpoint_by_val(&instance, "GET", "/random", NULL, 0, &callback_random, NULL);
    ulfius_add_endpoint_by_val(&instance, "GET", "/random/bytes", NULL, 0, &callback_random_bytes, NULL);
    
    // Default 404 handler
    ulfius_set_default_endpoint(&instance, &callback_default, NULL);
    
    // Start the server
    printf("🎲 Random Number Generator API\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("🚀 Server starting on http://localhost:%d\n", port);
    printf("📖 Endpoints:\n");
    printf("   • GET /              - API info\n");
    printf("   • GET /random        - Get random numbers\n");
    printf("   • GET /random/bytes  - Get random bytes\n");
    printf("   • GET /health        - Health check\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("Press Ctrl+C to stop\n\n");
    
    if (ulfius_start_framework(&instance) == U_OK) {
        printf("✅ Server running on port %d\n", port);
        
        // Wait for signal
        while (1) {
            sleep(1);
        }
    } else {
        fprintf(stderr, "❌ Error starting server on port %d\n", port);
        ulfius_clean_instance(&instance);
        return 1;
    }
    
    // Cleanup
    ulfius_stop_framework(&instance);
    ulfius_clean_instance(&instance);
    
    printf("👋 Server stopped\n");
    return 0;
}
