---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 09:31:16 EST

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
| CPU Cores (start) | 81 |
| CPU Cores (end) | 70 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 77 |
| Sample Rate | 1.28/sec |
| Health Score | 80% |
| Threads | 11 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 8 |
| Sample Rate | 0.13/sec |
| Health Score | 8% |
| Threads | 7 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (3 unique values: 70-81 cores)</summary>

```
1796912802 81
1796912807 81
1796912812 81
1796912817 81
1796912822 81
1796912827 81
1796912832 81
1796912837 81
1796912842 81
1796912847 81
1796912852 81
1796912857 81
1796912862 81
1796912867 81
1796912872 81
1796912877 81
1796912882 72
1796912887 72
1796912892 72
1796912897 72
```
</details>

---

