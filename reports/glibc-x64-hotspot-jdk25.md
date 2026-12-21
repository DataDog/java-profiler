---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-21 08:27:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 50 |
| CPU Cores (end) | 41 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 68 |
| Sample Rate | 1.13/sec |
| Health Score | 71% |
| Threads | 8 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 9 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (2 unique values: 41-50 cores)</summary>

```
1797859377 50
1797859382 50
1797859387 50
1797859392 41
1797859397 41
1797859402 41
1797859407 41
1797859412 41
1797859417 41
1797859422 41
1797859427 41
1797859432 41
1797859437 41
1797859442 41
1797859447 41
1797859452 41
1797859457 41
1797859462 41
1797859467 41
1797859472 41
```
</details>

---

