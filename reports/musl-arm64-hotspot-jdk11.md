---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-27 00:05:26 EST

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
| CPU Cores (start) | 14 |
| CPU Cores (end) | 14 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 95 |
| Sample Rate | 1.58/sec |
| Health Score | 99% |
| Threads | 8 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 11 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (1 unique values: 14-14 cores)</summary>

```
1798347678 14
1798347683 14
1798347688 14
1798347693 14
1798347698 14
1798347703 14
1798347708 14
1798347713 14
1798347718 14
1798347723 14
1798347728 14
1798347733 14
1798347738 14
1798347743 14
1798347748 14
1798347753 14
1798347758 14
1798347763 14
1798347768 14
1798347773 14
```
</details>

---

