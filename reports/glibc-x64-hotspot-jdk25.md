---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-17 10:27:32 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 87 |
| CPU Cores (end) | 78 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 76 |
| Sample Rate | 1.27/sec |
| Health Score | 79% |
| Threads | 12 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 6 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (4 unique values: 73-89 cores)</summary>

```
1797520888 87
1797520893 87
1797520898 87
1797520903 87
1797520908 87
1797520913 89
1797520918 89
1797520923 89
1797520928 89
1797520933 89
1797520938 89
1797520943 89
1797520948 89
1797520953 89
1797520958 73
1797520963 73
1797520968 73
1797520973 73
1797520978 73
1797520983 73
```
</details>

---

