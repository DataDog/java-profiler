---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 17:49:51 EST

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
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 75 |
| Sample Rate | 1.25/sec |
| Health Score | 78% |
| Threads | 9 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 10 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (2 unique values: 47-64 cores)</summary>

```
1796856355 47
1796856360 47
1796856365 47
1796856370 64
1796856375 64
1796856380 64
1796856385 64
1796856390 64
1796856395 64
1796856400 64
1796856405 64
1796856410 64
1796856415 64
1796856420 64
1796856425 64
1796856430 64
1796856435 64
1796856440 64
1796856445 64
1796856450 64
```
</details>

---

