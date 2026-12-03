---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-03 10:35:00 EST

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
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 100 |
| Sample Rate | 1.67/sec |
| Health Score | 104% |
| Threads | 10 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 35 |
| Sample Rate | 0.58/sec |
| Health Score | 36% |
| Threads | 9 |
| Allocations | 28 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796311712 64
1796311717 64
1796311722 64
1796311727 64
1796311732 64
1796311737 64
1796311742 64
1796311747 64
1796311752 64
1796311757 64
1796311762 64
1796311767 64
1796311772 64
1796311777 64
1796311783 64
1796311788 64
1796311793 64
1796311798 64
1796311803 64
1796311808 64
```
</details>

---

