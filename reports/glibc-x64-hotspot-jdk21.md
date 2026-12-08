---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 11:30:58 EST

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
| CPU Cores (start) | 25 |
| CPU Cores (end) | 23 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1302 |
| Sample Rate | 21.70/sec |
| Health Score | 1356% |
| Threads | 13 |
| Allocations | 845 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1436 |
| Sample Rate | 23.93/sec |
| Health Score | 1496% |
| Threads | 16 |
| Allocations | 893 |

<details>
<summary>CPU Timeline (3 unique values: 23-32 cores)</summary>

```
1796747126 25
1796747131 25
1796747136 25
1796747141 32
1796747146 32
1796747151 23
1796747156 23
1796747161 23
1796747166 23
1796747171 23
1796747176 23
1796747181 23
1796747186 23
1796747191 23
1796747196 23
1796747201 23
1796747206 23
1796747211 23
1796747216 23
1796747221 23
```
</details>

---

