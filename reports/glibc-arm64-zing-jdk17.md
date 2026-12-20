---
layout: default
title: glibc-arm64-zing-jdk17
---

## glibc-arm64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-20 14:06:41 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 9 |
| CPU Cores (end) | 14 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 117 |
| Sample Rate | 1.95/sec |
| Health Score | 122% |
| Threads | 8 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 7 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (2 unique values: 9-14 cores)</summary>

```
1797793402 9
1797793407 9
1797793412 9
1797793417 9
1797793422 9
1797793427 9
1797793432 9
1797793437 9
1797793442 9
1797793447 9
1797793452 14
1797793457 14
1797793462 14
1797793467 14
1797793472 14
1797793477 14
1797793482 14
1797793487 14
1797793492 14
1797793497 14
```
</details>

---

