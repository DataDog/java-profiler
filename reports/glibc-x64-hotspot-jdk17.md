---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 19:50:07 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 60 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 109 |
| Sample Rate | 1.82/sec |
| Health Score | 114% |
| Threads | 12 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 5 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (3 unique values: 46-60 cores)</summary>

```
1796777105 46
1796777110 46
1796777115 46
1796777120 46
1796777125 46
1796777130 46
1796777135 46
1796777140 46
1796777145 46
1796777150 51
1796777155 51
1796777160 51
1796777165 51
1796777170 51
1796777175 51
1796777180 51
1796777185 51
1796777190 51
1796777195 51
1796777200 51
```
</details>

---

