---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 11:23:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 29 |
| CPU Cores (end) | 28 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 124 |
| Sample Rate | 2.07/sec |
| Health Score | 129% |
| Threads | 10 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 5 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (4 unique values: 28-38 cores)</summary>

```
1797956140 29
1797956145 38
1797956150 38
1797956155 29
1797956160 29
1797956165 29
1797956170 29
1797956175 29
1797956180 29
1797956185 29
1797956190 29
1797956195 29
1797956200 29
1797956205 29
1797956210 29
1797956215 33
1797956220 33
1797956225 33
1797956230 33
1797956235 33
```
</details>

---

