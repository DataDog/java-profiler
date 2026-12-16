---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 05:53:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 68 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 150 |
| Sample Rate | 2.50/sec |
| Health Score | 156% |
| Threads | 10 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 10 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (2 unique values: 66-68 cores)</summary>

```
1797418165 68
1797418170 68
1797418175 68
1797418180 68
1797418185 68
1797418190 68
1797418195 68
1797418200 68
1797418205 66
1797418210 66
1797418215 66
1797418220 66
1797418225 66
1797418230 66
1797418235 66
1797418240 66
1797418245 66
1797418250 66
1797418255 66
1797418260 66
```
</details>

---

