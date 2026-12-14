---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-14 15:49:21 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 33 |
| CPU Cores (end) | 13 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 84 |
| Sample Rate | 1.40/sec |
| Health Score | 87% |
| Threads | 11 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 9 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (4 unique values: 13-64 cores)</summary>

```
1797281124 33
1797281129 33
1797281134 33
1797281139 33
1797281144 33
1797281149 33
1797281154 33
1797281159 33
1797281164 33
1797281169 64
1797281174 64
1797281179 64
1797281184 64
1797281189 64
1797281194 64
1797281199 64
1797281204 64
1797281209 64
1797281214 44
1797281219 44
```
</details>

---

