---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-10 11:50:04 EST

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
| CPU Cores (start) | 72 |
| CPU Cores (end) | 83 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 10 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (4 unique values: 72-85 cores)</summary>

```
1796921126 72
1796921131 72
1796921136 73
1796921141 73
1796921146 73
1796921151 73
1796921156 73
1796921161 73
1796921166 73
1796921171 73
1796921176 73
1796921181 73
1796921186 73
1796921191 76
1796921196 76
1796921201 76
1796921206 76
1796921211 76
1796921216 76
1796921221 76
```
</details>

---

