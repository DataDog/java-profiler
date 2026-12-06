---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-06 00:04:48 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 33 |
| CPU Cores (end) | 36 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 111 |
| Sample Rate | 1.85/sec |
| Health Score | 116% |
| Threads | 10 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 5 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (2 unique values: 33-36 cores)</summary>

```
1796533214 33
1796533219 33
1796533224 33
1796533229 33
1796533234 33
1796533239 33
1796533245 33
1796533250 33
1796533255 33
1796533260 33
1796533265 33
1796533270 33
1796533275 33
1796533280 33
1796533285 33
1796533290 33
1796533295 33
1796533300 33
1796533305 36
1796533310 36
```
</details>

---

