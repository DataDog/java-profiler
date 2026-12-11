---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 08:31:06 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 18 |
| CPU Cores (end) | 10 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 93 |
| Sample Rate | 1.55/sec |
| Health Score | 97% |
| Threads | 10 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 8 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (3 unique values: 10-30 cores)</summary>

```
1796995601 18
1796995606 18
1796995611 18
1796995616 18
1796995621 18
1796995626 18
1796995631 18
1796995636 18
1796995641 18
1796995646 18
1796995651 18
1796995656 18
1796995661 18
1796995666 30
1796995671 30
1796995676 30
1796995681 30
1796995686 30
1796995691 30
1796995696 30
```
</details>

---

