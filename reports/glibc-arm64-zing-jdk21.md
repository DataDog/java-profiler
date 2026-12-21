---
layout: default
title: glibc-arm64-zing-jdk21
---

## glibc-arm64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-20 20:33:34 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | zing |
| Java | jdk21 |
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
| CPU Samples | 141 |
| Sample Rate | 2.35/sec |
| Health Score | 147% |
| Threads | 8 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 58 |
| Sample Rate | 0.97/sec |
| Health Score | 61% |
| Threads | 11 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (2 unique values: 25-30 cores)</summary>

```
1797816609 25
1797816614 25
1797816619 25
1797816624 25
1797816629 25
1797816634 25
1797816639 30
1797816644 30
1797816649 30
1797816654 30
1797816659 30
1797816664 30
1797816669 30
1797816674 30
1797816679 30
1797816684 30
1797816689 30
1797816694 30
1797816699 30
1797816704 30
```
</details>

---

