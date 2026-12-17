---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-17 12:58:09 EST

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
| CPU Cores (start) | 43 |
| CPU Cores (end) | 40 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 69 |
| Sample Rate | 1.15/sec |
| Health Score | 72% |
| Threads | 9 |
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 9 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (5 unique values: 40-50 cores)</summary>

```
1797529898 43
1797529903 43
1797529908 43
1797529913 43
1797529918 43
1797529923 43
1797529928 43
1797529933 43
1797529938 43
1797529943 41
1797529948 41
1797529953 41
1797529958 50
1797529963 50
1797529968 50
1797529973 50
1797529978 50
1797529983 50
1797529988 50
1797529993 50
```
</details>

---

