---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 13:39:53 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 59 |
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
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 34 |
| Sample Rate | 0.57/sec |
| Health Score | 36% |
| Threads | 11 |
| Allocations | 28 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1796841402 64
1796841407 64
1796841412 59
1796841417 59
1796841422 59
1796841427 59
1796841432 59
1796841437 59
1796841442 59
1796841447 59
1796841452 59
1796841457 59
1796841462 59
1796841467 59
1796841472 59
1796841477 59
1796841482 59
1796841487 59
1796841492 59
1796841497 59
```
</details>

---

