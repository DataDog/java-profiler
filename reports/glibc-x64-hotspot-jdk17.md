---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-14 19:28:27 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 84 |
| CPU Cores (end) | 78 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 120 |
| Sample Rate | 2.00/sec |
| Health Score | 125% |
| Threads | 12 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 8 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (4 unique values: 76-87 cores)</summary>

```
1797294176 84
1797294181 84
1797294186 84
1797294191 87
1797294196 87
1797294201 78
1797294206 78
1797294211 78
1797294216 78
1797294221 78
1797294226 76
1797294231 76
1797294236 76
1797294241 76
1797294246 76
1797294251 76
1797294256 76
1797294261 76
1797294266 76
1797294271 76
```
</details>

---

