/*
 * test_net_host_validation.c — TRAPEZE-1: the URL host/port end up in a
 * command line run through system() by fetch_url(), so the parser must
 * refuse anything outside [A-Za-z0-9.-] for the host and digits for the port.
 *
 * Build/run: cc -std=c99 -Isrc tests/test_net_host_validation.c src/net.c \
 *               -o /tmp/t && /tmp/t
 */
#include <stdio.h>
#include <string.h>
#include "../src/net.h"

static int failures = 0;

static void expect_refused(const char *url)
{
    char scheme[16], host[256], path[512];
    int port = 0;
    int rc = trapeze_parse_url(url, scheme, sizeof(scheme), host,
                               sizeof(host), &port, path, sizeof(path));
    if (rc != -1) {
        fprintf(stderr, "  FAIL: %s accepted (host=\"%s\"), expected -1\n",
                url, host);
        failures++;
    }
}

static void expect_accepted(const char *url, const char *want_host)
{
    char scheme[16], host[256], path[512];
    int port = 0;
    int rc = trapeze_parse_url(url, scheme, sizeof(scheme), host,
                               sizeof(host), &port, path, sizeof(path));
    if (rc != 0) {
        fprintf(stderr, "  FAIL: %s refused, expected accept\n", url);
        failures++;
    } else if (strcmp(host, want_host) != 0) {
        fprintf(stderr, "  FAIL: %s host=\"%s\" expected \"%s\"\n",
                url, host, want_host);
        failures++;
    }
}

int main(void)
{
    printf("parse_url — shell metacharacters in host are refused\n");
    expect_refused("https://example.com;touch${IFS}/tmp/pwned/x");
    expect_refused("https://a;reboot/x");
    expect_refused("https://a|b/x");
    expect_refused("https://a&b/x");
    expect_refused("https://a$(id)/x");
    expect_refused("https://a`id`/x");
    expect_refused("https://a>out/x");
    expect_refused("https://a<in/x");
    expect_refused("https://a\"b/x");
    expect_refused("https://a'b/x");
    expect_refused("https://a b/x");
    expect_refused("https://a\nb/x");
    expect_refused("https://a%b/x");
    printf("parse_url — non-digit ports are refused\n");
    expect_refused("https://example.com:443abc/x");
    expect_refused("https://example.com:44;id/x");
    expect_refused("https://example.com:/x");
    printf("parse_url — normal hosts still accepted\n");
    expect_accepted("https://example.com/", "example.com");
    expect_accepted("https://sub-domain.example.org:8443/x", "sub-domain.example.org");
    expect_accepted("https://192.168.1.100:8080/f.pdf", "192.168.1.100");

    if (failures) { fprintf(stderr, "%d failure(s)\n", failures); return 1; }
    printf("all passed\n");
    return 0;
}
