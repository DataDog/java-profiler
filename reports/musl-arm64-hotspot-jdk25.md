---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-21 13:31:07 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 18 |
| CPU Cores (end) | 10 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 82 |
| Sample Rate | 1.37/sec |
| Health Score | 86% |
| Threads | 10 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 6 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (3 unique values: 10-30 cores)</summary>

```
1797877454 18
1797877459 18
1797877464 18
1797877469 18
1797877474 18
1797877479 18
1797877484 18
1797877489 18
1797877494 18
1797877499 18
1797877504 18
1797877509 18
1797877514 30
1797877519 30
1797877524 30
1797877529 30
1797877534 30
1797877539 30
1797877544 30
1797877549 30
```
</details>

---

