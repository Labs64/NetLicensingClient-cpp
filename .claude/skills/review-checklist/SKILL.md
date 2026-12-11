---
name: review-checklist
description: Use when reviewing a change to the NetLicensing C++ client (NetLicensingClient-cpp) - lists its risk areas, compatibility promises and recurring defects to check in every review.
---

# Review checklist: NetLicensing C++ client

The source of truth for the API is the OpenAPI spec:
https://netlicensing.io/NetLicensing-API/v2.x/netlicensing.yaml. Check names, paths, enum values, roles and error
ids against it, not against memory or another client.

## Security model

- `Context` security mode decides the credentials: `BASIC_AUTHENTICATION`, `APIKEY_IDENTIFICATION` (user `apiKey`)
  or `ANONYMOUS_IDENTIFICATION`.
- Signatures: NetLicensing signs only XML validation responses. This client does not verify signatures, so it must
  not claim that a file is checked or checkable offline. Adding verification is a security decision: check the
  signature algorithm rules, one `Signature`, the reference, and that only the configured public key is trusted.
- Never commit private keys or real API keys.

## Compatibility promises

- The library builds as C++14; the tests are C++17. Public headers must compile with GCC, Clang and MSVC, and must
  not leak system macros (`STATUS`, `CURRENCY`, ...).
- Every error is a `RestException` (NetLicensing answered with an error), a `ServiceException` (no answer) or a
  `MalformedArgumentsException`. A response of the wrong shape must not throw a jsoncpp exception: the traversal
  helpers in `traversal.h` treat it as missing.
- Any change a caller can observe goes into the GitHub release notes under "Behaviour change".

## API contracts that are easy to get wrong

- A missing entity is HTTP 400 with `NotFoundException`, not 404.
- Every unknown form field becomes a custom property on the server. Converters send only fields the caller set
  (or that were read from the server): never give a field a default that `toParametersList` would send. Server-owned
  properties (`inUse`, `productModuleName`) are not sent back.
- Unknown enum values from the server map to `UNKNOWN` and are never sent back.
- Bundles and notifications have no `forceCascade`; transactions cannot be deleted.
- `sendOrderConfirmation` sends a real e-mail: never call it in tests or the demo.

## Recurring defects

- A getter that returns a default for an unset field hides whether it was set: keep `isXSet()` next to it.
- A stack buffer handed to libcurl (`CURLOPT_ERRORBUFFER`) must be unset before the function returns.
- The demo must record every number it creates before the next call, and exit non-zero when a cleanup fails.
