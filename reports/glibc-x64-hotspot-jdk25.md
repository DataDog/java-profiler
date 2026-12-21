---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-21 13:19:37 EST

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
| CPU Cores (start) | 23 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 79 |
| Sample Rate | 1.32/sec |
| Health Score | 82% |
| Threads | 10 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 10 |
| Sample Rate | 0.17/sec |
| Health Score | 11% |
| Threads | 6 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (2 unique values: 23-32 cores)</summary>

```
1797876790 23
1797876795 23
1797876800 23
1797876805 23
1797876810 23
1797876815 23
1797876820 23
1797876825 23
1797876830 23
1797876835 23
1797876840 23
1797876845 32
1797876850 32
1797876855 32
1797876860 32
1797876865 32
1797876870 32
1797876875 32
1797876880 32
1797876885 32
```
</details>

---

