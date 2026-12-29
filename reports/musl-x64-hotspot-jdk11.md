---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-29 18:51:49 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 61 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 119 |
| Sample Rate | 1.98/sec |
| Health Score | 124% |
| Threads | 10 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 7 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (4 unique values: 61-96 cores)</summary>

```
1798588053 61
1798588058 61
1798588063 61
1798588068 61
1798588073 61
1798588078 61
1798588083 61
1798588088 61
1798588093 61
1798588098 61
1798588103 70
1798588108 70
1798588113 70
1798588118 70
1798588123 70
1798588128 70
1798588133 87
1798588138 87
1798588143 87
1798588148 87
```
</details>

---

