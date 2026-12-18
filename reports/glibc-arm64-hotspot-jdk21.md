---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-18 10:41:04 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 90 |
| Sample Rate | 1.50/sec |
| Health Score | 94% |
| Threads | 11 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 5 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (2 unique values: 46-64 cores)</summary>

```
1797608260 46
1797608265 46
1797608270 46
1797608275 46
1797608280 64
1797608285 64
1797608290 64
1797608295 64
1797608300 64
1797608305 64
1797608310 64
1797608315 64
1797608320 64
1797608325 64
1797608330 64
1797608335 64
1797608340 64
1797608345 64
1797608350 64
1797608355 64
```
</details>

---

