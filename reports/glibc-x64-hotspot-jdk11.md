---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-22 06:01:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 67 |
| CPU Cores (end) | 83 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 127 |
| Sample Rate | 2.12/sec |
| Health Score | 132% |
| Threads | 9 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 8 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (5 unique values: 67-83 cores)</summary>

```
1797936918 67
1797936923 69
1797936928 69
1797936933 71
1797936938 71
1797936943 71
1797936948 71
1797936953 74
1797936958 74
1797936963 74
1797936968 74
1797936973 74
1797936978 74
1797936983 74
1797936988 74
1797936993 74
1797936998 74
1797937003 74
1797937008 74
1797937013 74
```
</details>

---

