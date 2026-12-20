#define _CRT_SECURE_NO_WARNINGS
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "github_parse.h"

static const char *FindKey(const char *json, const char *key)
{
    char needle[96];
    _snprintf(needle, sizeof(needle), "\"%s\"", key);
    const char *p = json;
    while ((p = strstr(p, needle)) != NULL)
    {
        p += strlen(needle);
        while (*p && isspace((unsigned char)*p))
            p++;
        if (*p == ':')
            return p + 1;
        p++;
    }
    return NULL;
}

static int HexDigit(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

static int AppendUtf8(char *out, int outSize, int *n, uint32_t cp)
{
    if (cp <= 0x7f)
    {
        if (*n + 1 >= outSize)
            return 0;
        out[(*n)++] = (char)cp;
    }
    else if (cp <= 0x7ff)
    {
        if (*n + 2 >= outSize)
            return 0;
        out[(*n)++] = (char)(0xc0 | (cp >> 6));
        out[(*n)++] = (char)(0x80 | (cp & 0x3f));
    }
    else if (cp <= 0xffff)
    {
        if (*n + 3 >= outSize)
            return 0;
        out[(*n)++] = (char)(0xe0 | (cp >> 12));
        out[(*n)++] = (char)(0x80 | ((cp >> 6) & 0x3f));
        out[(*n)++] = (char)(0x80 | (cp & 0x3f));
    }
    else
    {
        if (*n + 4 >= outSize)
            return 0;
        out[(*n)++] = (char)(0xf0 | (cp >> 18));
        out[(*n)++] = (char)(0x80 | ((cp >> 12) & 0x3f));
        out[(*n)++] = (char)(0x80 | ((cp >> 6) & 0x3f));
        out[(*n)++] = (char)(0x80 | (cp & 0x3f));
    }
    return 1;
}

static int ReadHex4(const char **p, uint32_t *cp)
{
    uint32_t v = 0;
    for (int i = 0; i < 4; i++)
    {
        int d = HexDigit(*(*p)++);
        if (d < 0)
            return 0;
        v = (v << 4) | (uint32_t)d;
    }
    *cp = v;
    return 1;
}

static int JsonString(const char *json, const char *key, char *out, int outSize)
{
    const char *p = FindKey(json, key);
    if (!p)
        return 0;
    while (*p && isspace((unsigned char)*p))
        p++;
    if (*p++ != '"')
        return 0;

    int n = 0;
    while (*p && *p != '"')
    {
        unsigned char c = (unsigned char)*p++;
        if (c != '\\')
        {
            if (n + 1 >= outSize)
                return 0;
            out[n++] = (char)c;
            continue;
        }
        if (!*p)
            return 0;
        char esc = *p++;
        switch (esc)
        {
        case '"':
        case '\\':
        case '/':
            if (n + 1 >= outSize)
                return 0;
            out[n++] = esc;
            break;
        case 'b':
            if (n + 1 >= outSize)
                return 0;
            out[n++] = '\b';
            break;
        case 'f':
            if (n + 1 >= outSize)
                return 0;
            out[n++] = '\f';
            break;
        case 'n':
            if (n + 1 >= outSize)
                return 0;
            out[n++] = '\n';
            break;
        case 'r':
            if (n + 1 >= outSize)
                return 0;
            out[n++] = '\r';
            break;
        case 't':
            if (n + 1 >= outSize)
                return 0;
            out[n++] = '\t';
            break;
        case 'u':
        {
            uint32_t cp;
            if (!ReadHex4(&p, &cp))
                return 0;
            if (cp >= 0xd800 && cp <= 0xdbff)
            {
                uint32_t low;
                if (p[0] != '\\' || p[1] != 'u')
                    return 0;
                p += 2;
                if (!ReadHex4(&p, &low) || low < 0xdc00 || low > 0xdfff)
                    return 0;
                cp = 0x10000 + ((cp - 0xd800) << 10) + (low - 0xdc00);
            }
            if (!AppendUtf8(out, outSize, &n, cp))
                return 0;
            break;
        }
        default:
            return 0;
        }
    }
    if (*p != '"')
        return 0;
    out[n] = 0;
    return 1;
}

static int JsonNumber(const char *json, const char *key, int *out)
{
    const char *p = FindKey(json, key);
    if (!p)
        return 0;
    while (*p && isspace((unsigned char)*p))
        p++;
    char *end = NULL;
    long value = strtol(p, &end, 10);
    if (end == p || value < 0 || value > 2147483647L)
        return 0;
    *out = (int)value;
    return 1;
}

int GitHubParseRepositoryJson(const char *json, GitHubParsedData *out)
{
    if (!json || !out)
        return 0;
    memset(out, 0, sizeof(*out));
    if (!JsonString(json, "full_name", out->fullName, sizeof(out->fullName)))
        return 0;
    JsonString(json, "description", out->description, sizeof(out->description));
    JsonString(json, "language", out->language, sizeof(out->language));
    JsonString(json, "html_url", out->htmlUrl, sizeof(out->htmlUrl));
    JsonString(json, "updated_at", out->updatedAt, sizeof(out->updatedAt));
    JsonNumber(json, "stargazers_count", &out->stars);
    JsonNumber(json, "forks_count", &out->forks);
    JsonNumber(json, "open_issues_count", &out->issues);
    return 1;
}

static int ParseInt(const char *p, int *out)
{
    char *end = NULL;
    long value = strtol(p, &end, 10);
    if (end == p || value < 0 || value > 4)
        return 0;
    *out = (int)value;
    return 1;
}

int GitHubParseContributionHtml(const char *html, GitHubContributionData *out)
{
    if (!html || !out)
        return 0;
    memset(out, 0, sizeof(*out));
    const char *p = html;
    while (out->count < GITHUB_CONTRIBUTION_MAX)
    {
        const char *date = strstr(p, "data-date=\"");
        if (!date)
            break;
        date += 11;
        const char *level = strstr(date, "data-level=\"");
        if (!level)
            break;
        const char *nextDate = strstr(date, "data-date=\"");
        if (nextDate && level > nextDate)
        {
            p = nextDate;
            continue;
        }
        level += 12;
        int value;
        if (!ParseInt(level, &value))
        {
            p = date;
            continue;
        }
        out->level[out->count++] = value;
        p = date;
    }
    return out->count > 0;
}
