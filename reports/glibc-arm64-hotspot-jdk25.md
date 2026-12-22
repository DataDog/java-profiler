---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-22 05:56:44 EST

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
| CPU Samples | 80 |
| Sample Rate | 1.33/sec |
| Health Score | 83% |
| Threads | 10 |
| Allocations | 81 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 10 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1797936728 64
1797936733 64
1797936738 64
1797936743 64
1797936748 64
1797936753 64
1797936758 64
1797936763 64
1797936768 64
1797936773 64
1797936778 64
1797936783 64
1797936788 64
1797936793 64
1797936798 64
1797936803 64
1797936808 64
1797936813 64
1797936818 64
1797936823 64
```
</details>

---

