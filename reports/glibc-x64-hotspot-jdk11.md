---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 22:46:39 EST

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
| CPU Cores (start) | 37 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 10 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 6 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (3 unique values: 37-70 cores)</summary>

```
1797478898 37
1797478903 37
1797478908 37
1797478913 37
1797478918 37
1797478923 37
1797478928 70
1797478933 70
1797478938 70
1797478943 70
1797478948 70
1797478953 70
1797478958 70
1797478963 70
1797478968 70
1797478973 70
1797478978 70
1797478983 70
1797478988 70
1797478993 70
```
</details>

---

