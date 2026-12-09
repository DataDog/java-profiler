---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 11:27:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 90 |
| Sample Rate | 1.50/sec |
| Health Score | 94% |
| Threads | 9 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 32 |
| Sample Rate | 0.53/sec |
| Health Score | 33% |
| Threads | 10 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (3 unique values: 42-59 cores)</summary>

```
1796833320 47
1796833325 47
1796833330 47
1796833335 47
1796833340 47
1796833345 42
1796833350 42
1796833355 42
1796833360 42
1796833365 42
1796833370 42
1796833375 42
1796833380 42
1796833385 47
1796833390 47
1796833395 47
1796833400 47
1796833405 47
1796833410 47
1796833415 47
```
</details>

---

