---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-07 06:31:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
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
| CPU Samples | 84 |
| Sample Rate | 1.40/sec |
| Health Score | 87% |
| Threads | 9 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 829 |
| Sample Rate | 13.82/sec |
| Health Score | 864% |
| Threads | 10 |
| Allocations | 492 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796642793 64
1796642798 64
1796642803 64
1796642808 64
1796642813 64
1796642818 64
1796642823 64
1796642828 64
1796642833 64
1796642838 64
1796642843 64
1796642848 64
1796642853 64
1796642858 64
1796642863 64
1796642868 64
1796642873 64
1796642878 64
1796642883 64
1796642888 64
```
</details>

---

