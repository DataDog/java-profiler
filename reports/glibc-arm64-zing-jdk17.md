---
layout: default
title: glibc-arm64-zing-jdk17
---

## glibc-arm64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-22 00:03:38 EST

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
| CPU Cores (start) | 25 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 151 |
| Sample Rate | 2.52/sec |
| Health Score | 158% |
| Threads | 8 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 40 |
| Sample Rate | 0.67/sec |
| Health Score | 42% |
| Threads | 8 |
| Allocations | 31 |

<details>
<summary>CPU Timeline (3 unique values: 20-30 cores)</summary>

```
1797915621 25
1797915626 25
1797915631 25
1797915636 20
1797915641 20
1797915646 20
1797915651 20
1797915656 20
1797915661 20
1797915666 25
1797915671 25
1797915676 25
1797915681 25
1797915686 25
1797915691 25
1797915696 25
1797915701 30
1797915706 30
1797915711 30
1797915716 30
```
</details>

---

