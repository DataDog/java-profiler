---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 16:11:01 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 75 |
| CPU Cores (end) | 82 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 177 |
| Sample Rate | 2.95/sec |
| Health Score | 184% |
| Threads | 10 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 68 |
| Sample Rate | 1.13/sec |
| Health Score | 71% |
| Threads | 10 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (3 unique values: 75-82 cores)</summary>

```
1797627925 75
1797627930 75
1797627935 75
1797627940 75
1797627945 75
1797627950 75
1797627955 75
1797627960 75
1797627965 75
1797627970 75
1797627975 75
1797627980 75
1797627985 77
1797627990 77
1797627995 77
1797628000 77
1797628006 77
1797628011 77
1797628016 77
1797628021 77
```
</details>

---

