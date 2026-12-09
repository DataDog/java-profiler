---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-08 19:42:30 EST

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
| CPU Cores (start) | 32 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 93 |
| Sample Rate | 1.55/sec |
| Health Score | 97% |
| Threads | 9 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 8 |
| Allocations | 27 |

<details>
<summary>CPU Timeline (2 unique values: 32-44 cores)</summary>

```
1796776694 32
1796776699 32
1796776704 32
1796776709 32
1796776714 32
1796776719 32
1796776724 32
1796776729 32
1796776734 32
1796776739 32
1796776744 32
1796776749 32
1796776754 44
1796776759 44
1796776764 44
1796776769 44
1796776774 44
1796776779 44
1796776784 44
1796776789 44
```
</details>

---

