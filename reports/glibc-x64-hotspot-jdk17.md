---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-15 14:55:33 EST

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
| CPU Cores (start) | 82 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 117 |
| Sample Rate | 1.95/sec |
| Health Score | 122% |
| Threads | 8 |
| Allocations | 44 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 6 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (4 unique values: 82-92 cores)</summary>

```
1797364163 82
1797364168 82
1797364173 82
1797364178 82
1797364183 82
1797364188 82
1797364193 82
1797364198 82
1797364203 82
1797364208 90
1797364213 90
1797364218 90
1797364223 90
1797364228 90
1797364233 90
1797364238 90
1797364243 90
1797364248 92
1797364253 92
1797364258 92
```
</details>

---

