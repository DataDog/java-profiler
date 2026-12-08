---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 11:30:58 EST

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
| CPU Cores (start) | 85 |
| CPU Cores (end) | 85 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1127 |
| Sample Rate | 18.78/sec |
| Health Score | 1174% |
| Threads | 13 |
| Allocations | 841 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1507 |
| Sample Rate | 25.12/sec |
| Health Score | 1570% |
| Threads | 19 |
| Allocations | 891 |

<details>
<summary>CPU Timeline (2 unique values: 85-87 cores)</summary>

```
1796747110 85
1796747115 85
1796747120 85
1796747125 85
1796747130 85
1796747135 85
1796747140 85
1796747145 85
1796747150 85
1796747155 87
1796747160 87
1796747165 87
1796747170 87
1796747175 87
1796747180 87
1796747185 87
1796747190 85
1796747195 85
1796747200 85
1796747205 85
```
</details>

---

