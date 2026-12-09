---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 18:39:52 EST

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
| CPU Cores (start) | 28 |
| CPU Cores (end) | 63 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 12 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 7 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (3 unique values: 28-63 cores)</summary>

```
1796859191 28
1796859196 28
1796859201 28
1796859206 28
1796859211 28
1796859216 28
1796859221 28
1796859226 28
1796859231 28
1796859236 28
1796859241 28
1796859247 28
1796859252 28
1796859257 61
1796859262 61
1796859267 61
1796859272 61
1796859277 61
1796859282 61
1796859287 63
```
</details>

---

