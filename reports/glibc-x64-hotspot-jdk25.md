---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 09:08:58 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 80 |
| CPU Cores (end) | 72 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 76 |
| Sample Rate | 1.27/sec |
| Health Score | 79% |
| Threads | 9 |
| Allocations | 77 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 5 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (2 unique values: 72-80 cores)</summary>

```
1796997773 80
1796997778 80
1796997783 80
1796997788 80
1796997793 80
1796997798 80
1796997803 80
1796997808 80
1796997813 80
1796997818 72
1796997823 72
1796997828 72
1796997833 72
1796997838 72
1796997843 72
1796997848 72
1796997853 72
1796997858 72
1796997863 72
1796997868 72
```
</details>

---

