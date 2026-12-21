---
layout: default
title: glibc-x64-zing-jdk17
---

## glibc-x64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-21 13:35:25 EST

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
| CPU Cores (start) | 49 |
| CPU Cores (end) | 67 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 112 |
| Sample Rate | 1.87/sec |
| Health Score | 117% |
| Threads | 9 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 6 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 47-67 cores)</summary>

```
1797877893 49
1797877898 47
1797877903 47
1797877908 47
1797877913 47
1797877918 47
1797877923 47
1797877928 47
1797877933 47
1797877938 49
1797877943 49
1797877948 49
1797877953 49
1797877958 67
1797877963 67
1797877968 67
1797877973 67
1797877978 67
1797877983 67
1797877988 67
```
</details>

---

