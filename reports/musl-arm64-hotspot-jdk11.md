---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 00:03:02 EST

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
| CPU Cores (start) | 59 |
| CPU Cores (end) | 33 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 109 |
| Sample Rate | 1.82/sec |
| Health Score | 114% |
| Threads | 11 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 33 |
| Sample Rate | 0.55/sec |
| Health Score | 34% |
| Threads | 11 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (3 unique values: 33-64 cores)</summary>

```
1796878722 59
1796878727 64
1796878732 64
1796878737 64
1796878742 64
1796878747 64
1796878752 64
1796878757 64
1796878762 64
1796878767 64
1796878772 64
1796878777 64
1796878782 64
1796878788 64
1796878793 64
1796878798 33
1796878803 33
1796878808 33
1796878813 33
1796878818 33
```
</details>

---

