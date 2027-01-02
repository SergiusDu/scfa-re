// Mark the start of the trial executable before checking its linked answer.
#include <stdio.h>

int receipt_answer(void);

int main(
  void
)
{
  FILE* started = fopen("test.start", "ab");
  if (!started)
    return 1;
  const int mark = fputc(1, started);
  if (fclose(started) != 0 || mark == EOF)
    return 1;
  return receipt_answer() != 7;
}
