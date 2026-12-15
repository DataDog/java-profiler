---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-15 09:56:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 61 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 118 |
| Sample Rate | 1.97/sec |
| Health Score | 123% |
| Threads | 8 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 5 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (3 unique values: 61-66 cores)</summary>

```
1797346285 61
1797346290 61
1797346295 61
1797346300 63
1797346305 63
1797346310 63
1797346315 63
1797346320 63
1797346325 63
1797346330 63
1797346335 63
1797346340 63
1797346345 63
1797346350 63
1797346355 63
1797346360 63
1797346365 63
1797346370 63
1797346375 63
1797346380 63
```
</details>

---

