#ifndef PROMDOCK_GITHUB_PARSE_H
#define PROMDOCK_GITHUB_PARSE_H

#define GITHUB_CONTRIBUTION_MAX 371

typedef struct
{
    char fullName[128];
    char description[256];
    char language[32];
    char htmlUrl[512];
    char updatedAt[32];
    int stars;
    int forks;
    int issues;
} GitHubParsedData;

typedef struct
{
    int count;
    int level[GITHUB_CONTRIBUTION_MAX];
} GitHubContributionData;

int GitHubParseRepositoryJson(const char *json, GitHubParsedData *out);
int GitHubParseContributionHtml(const char *html, GitHubContributionData *out);

#endif
