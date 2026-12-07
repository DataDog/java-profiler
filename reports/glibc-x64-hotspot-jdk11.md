---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-07 06:52:59 EST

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
| CPU Cores (start) | 75 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 135 |
| Sample Rate | 2.25/sec |
| Health Score | 141% |
| Threads | 11 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (5 unique values: 72-79 cores)</summary>

```
1796644167 75
1796644172 76
1796644177 76
1796644182 76
1796644187 79
1796644192 79
1796644197 72
1796644202 72
1796644207 72
1796644212 72
1796644217 72
1796644222 72
1796644227 72
1796644232 72
1796644237 72
1796644242 72
1796644247 72
1796644252 72
1796644257 72
1796644263 74
```
</details>

---

