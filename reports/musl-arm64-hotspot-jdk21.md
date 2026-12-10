---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 13:00:26 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 36 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 97 |
| Sample Rate | 1.62/sec |
| Health Score | 101% |
| Threads | 12 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 9 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 36-46 cores)</summary>

```
1796925374 36
1796925379 36
1796925384 36
1796925389 36
1796925394 36
1796925399 36
1796925404 41
1796925409 41
1796925414 41
1796925419 41
1796925424 41
1796925429 41
1796925434 41
1796925439 41
1796925444 41
1796925449 41
1796925454 46
1796925459 46
1796925464 46
1796925469 46
```
</details>

---

