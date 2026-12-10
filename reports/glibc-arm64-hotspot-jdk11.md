---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 13:02:07 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 97 |
| Sample Rate | 1.62/sec |
| Health Score | 101% |
| Threads | 9 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 8 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796925373 64
1796925378 64
1796925383 64
1796925388 64
1796925393 64
1796925398 64
1796925403 64
1796925408 64
1796925413 64
1796925418 64
1796925423 64
1796925428 64
1796925433 64
1796925438 64
1796925443 64
1796925448 64
1796925453 64
1796925459 64
1796925464 64
1796925469 64
```
</details>

---

