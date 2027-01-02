/* Gives the game link one archive member whose contribution survives optimization. */
#ifndef SCFA_LINK_FIXTURE_FUNCTION
#define SCFA_LINK_FIXTURE_FUNCTION ScfaLinkFixtureValue
#endif
int SCFA_LINK_FIXTURE_FUNCTION(void);

int SCFA_LINK_FIXTURE_FUNCTION(void)
{
    static volatile int value;
    return value;
}
