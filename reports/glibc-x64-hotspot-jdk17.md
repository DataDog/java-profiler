---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-15 15:58:51 EST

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
| CPU Cores (start) | 73 |
| CPU Cores (end) | 72 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 9 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 7 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (3 unique values: 72-94 cores)</summary>

```
1797368079 73
1797368084 73
1797368089 94
1797368094 94
1797368099 72
1797368104 72
1797368109 72
1797368114 72
1797368119 72
1797368124 72
1797368129 72
1797368134 72
1797368139 72
1797368144 72
1797368149 72
1797368154 72
1797368159 72
1797368164 72
1797368169 72
1797368174 72
```
</details>

---

