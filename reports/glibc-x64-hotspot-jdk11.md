---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 07:06:46 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 65 |
| CPU Cores (end) | 63 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 145 |
| Sample Rate | 2.42/sec |
| Health Score | 151% |
| Threads | 11 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 12 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (2 unique values: 63-65 cores)</summary>

```
1796990392 65
1796990397 65
1796990402 65
1796990407 63
1796990412 63
1796990417 63
1796990422 63
1796990427 65
1796990432 65
1796990437 63
1796990442 63
1796990447 63
1796990452 63
1796990457 63
1796990462 63
1796990467 63
1796990472 63
1796990477 63
1796990482 63
1796990487 63
```
</details>

---

