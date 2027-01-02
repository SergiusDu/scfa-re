/* Checks that the game's link accounts for a library even when its function stays out of line. */
int ScfaLinkFixtureValue(void);
#if defined(SCFA_LINK_FIXTURE_SECOND)
int ScfaLinkFixtureSecondValue(void);
#endif

#if defined(_WIN32)
int ScfaLinkFixtureEntry(void);
int ScfaLinkFixtureEntry(void)
#else
int main(void)
#endif
{
#if defined(SCFA_LINK_FIXTURE_SECOND)
    return ScfaLinkFixtureValue() + ScfaLinkFixtureSecondValue();
#else
    return ScfaLinkFixtureValue();
#endif
}
