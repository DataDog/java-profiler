---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-15 15:58:53 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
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
| CPU Samples | 121 |
| Sample Rate | 2.02/sec |
| Health Score | 126% |
| Threads | 11 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 10 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (3 unique values: 72-94 cores)</summary>

```
1797368080 73
1797368085 73
1797368090 94
1797368095 94
1797368100 94
1797368105 72
1797368110 72
1797368115 72
1797368120 72
1797368125 72
1797368130 72
1797368135 72
1797368140 72
1797368145 72
1797368150 72
1797368155 72
1797368160 72
1797368165 72
1797368170 72
1797368175 72
```
</details>

---

