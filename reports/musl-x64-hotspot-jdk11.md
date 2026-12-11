---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 07:50:29 EST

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
| CPU Cores (start) | 48 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 133 |
| Sample Rate | 2.22/sec |
| Health Score | 139% |
| Threads | 9 |
| Allocations | 77 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 8 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (5 unique values: 47-57 cores)</summary>

```
1796993187 48
1796993192 48
1796993197 48
1796993202 48
1796993207 48
1796993212 48
1796993217 48
1796993222 48
1796993227 48
1796993232 48
1796993237 48
1796993242 50
1796993247 50
1796993252 50
1796993257 50
1796993262 49
1796993267 49
1796993272 47
1796993277 47
1796993282 47
```
</details>

---

