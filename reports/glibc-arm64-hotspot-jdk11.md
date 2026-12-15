---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-15 09:56:17 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 55 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 108 |
| Sample Rate | 1.80/sec |
| Health Score | 112% |
| Threads | 9 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 34 |
| Sample Rate | 0.57/sec |
| Health Score | 36% |
| Threads | 11 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (3 unique values: 55-64 cores)</summary>

```
1797346290 55
1797346295 55
1797346300 55
1797346305 55
1797346310 55
1797346315 55
1797346320 60
1797346325 60
1797346330 60
1797346335 60
1797346340 60
1797346345 64
1797346350 64
1797346355 64
1797346360 64
1797346365 64
1797346370 64
1797346375 64
1797346380 64
1797346385 64
```
</details>

---

