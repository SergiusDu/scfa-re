// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Each way in which code that reads the mouse could wait, and the refusal of the compiler that stands behind it.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#where-each-part-is-proven
struct GpuFence
{
  void Wait(); // expected-note{{declaration cannot be inferred 'nonblocking'}}
};

void CaptureWithWait(
  GpuFence& fence
) [[clang::nonblocking]]
{
  fence.Wait(); // expected-error{{function with 'nonblocking' attribute must not call non-'nonblocking' function}}
}

void CaptureWithUnknownCallback(
  void (*notify)(unsigned), // expected-note{{function pointer cannot be inferred 'nonblocking'}}
  const unsigned sequence
) [[clang::nonblocking]]
{
  notify(sequence); // expected-error{{function with 'nonblocking' attribute must not call non-'nonblocking' function}}
}

unsigned* CaptureWithAllocation(
  const unsigned sequence
) [[clang::nonblocking]]
{
  // expected-error@+1{{function with 'nonblocking' attribute must not allocate or deallocate memory}}
  return new unsigned(sequence);
}

struct CursorPixels
{
  virtual unsigned Read() const = 0; // expected-note{{cannot be inferred 'nonblocking'}}
};

unsigned CaptureWithUnresolvedPixelSource(
  const CursorPixels& source
) [[clang::nonblocking]]
{
  // expected-error@+1{{function with 'nonblocking' attribute must not call non-'nonblocking' function}}
  return source.Read();
}

struct PublishedInput
{
  unsigned sequence;
};

void CaptureValue(
  PublishedInput& output,
  const unsigned sequence
) [[clang::nonblocking]]
{
  output.sequence = sequence;
}
