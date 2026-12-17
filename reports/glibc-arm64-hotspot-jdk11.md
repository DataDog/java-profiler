---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 01:22:12 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 90 |
| Sample Rate | 1.50/sec |
| Health Score | 94% |
| Threads | 8 |
| Allocations | 48 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 10 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797488310 30
1797488315 30
1797488320 30
1797488325 30
1797488330 30
1797488335 30
1797488340 30
1797488345 30
1797488350 30
1797488355 30
1797488360 30
1797488365 30
1797488370 30
1797488375 30
1797488380 30
1797488385 30
1797488390 30
1797488395 30
1797488400 30
1797488405 30
```
</details>

---

