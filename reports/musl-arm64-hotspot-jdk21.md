---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-02 09:27:49 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 41 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 91 |
| Sample Rate | 1.52/sec |
| Health Score | 95% |
| Threads | 9 |
| Allocations | 81 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 9 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 41-64 cores)</summary>

```
1796221351 41
1796221356 41
1796221361 41
1796221366 41
1796221371 41
1796221376 41
1796221381 41
1796221386 41
1796221391 41
1796221396 41
1796221401 41
1796221406 46
1796221411 46
1796221416 46
1796221421 46
1796221426 46
1796221431 46
1796221436 46
1796221441 46
1796221447 46
```
</details>

---

