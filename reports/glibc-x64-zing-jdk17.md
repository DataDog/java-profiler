---
layout: default
title: glibc-x64-zing-jdk17
---

## glibc-x64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-16 12:59:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 40 |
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
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 8 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (5 unique values: 39-64 cores)</summary>

```
1797443757 40
1797443762 39
1797443767 39
1797443772 39
1797443777 39
1797443782 39
1797443787 39
1797443792 39
1797443797 39
1797443802 39
1797443807 39
1797443812 48
1797443817 48
1797443822 48
1797443827 48
1797443832 48
1797443837 48
1797443843 48
1797443848 48
1797443853 56
```
</details>

---

