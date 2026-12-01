---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-01 13:26:30 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 79 |
| CPU Cores (end) | 79 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 81 |
| Sample Rate | 1.35/sec |
| Health Score | 84% |
| Threads | 9 |
| Allocations | 38 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 9 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (2 unique values: 79-81 cores)</summary>

```
1796149310 79
1796149315 79
1796149320 79
1796149325 79
1796149330 81
1796149335 81
1796149340 81
1796149345 81
1796149350 81
1796149355 81
1796149360 81
1796149365 81
1796149370 81
1796149375 81
1796149380 81
1796149385 81
1796149390 81
1796149395 81
1796149400 81
1796149405 79
```
</details>

---

