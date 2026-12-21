---
layout: default
title: glibc-arm64-zing-jdk21
---

## glibc-arm64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-21 13:35:24 EST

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
| CPU Cores (start) | 47 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 114 |
| Sample Rate | 1.90/sec |
| Health Score | 119% |
| Threads | 7 |
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 7 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (2 unique values: 47-64 cores)</summary>

```
1797877922 47
1797877928 47
1797877933 47
1797877938 47
1797877943 47
1797877948 47
1797877953 47
1797877958 47
1797877963 47
1797877968 47
1797877973 47
1797877978 47
1797877983 47
1797877988 47
1797877993 47
1797877998 47
1797878003 47
1797878008 64
1797878013 64
1797878018 64
```
</details>

---

