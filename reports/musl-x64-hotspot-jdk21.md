---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 08:31:07 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 35 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 118 |
| Sample Rate | 1.97/sec |
| Health Score | 123% |
| Threads | 10 |
| Allocations | 86 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 7 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (4 unique values: 35-59 cores)</summary>

```
1796995574 59
1796995579 39
1796995584 39
1796995589 47
1796995594 47
1796995599 47
1796995604 47
1796995609 47
1796995614 47
1796995619 47
1796995624 47
1796995629 47
1796995634 47
1796995639 47
1796995644 47
1796995649 47
1796995654 47
1796995659 47
1796995664 47
1796995669 47
```
</details>

---

