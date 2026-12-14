---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-14 15:49:22 EST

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
| CPU Cores (start) | 21 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 113 |
| Sample Rate | 1.88/sec |
| Health Score | 117% |
| Threads | 11 |
| Allocations | 78 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 9 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (4 unique values: 21-38 cores)</summary>

```
1797281113 21
1797281118 21
1797281123 21
1797281128 21
1797281133 21
1797281138 21
1797281143 21
1797281148 38
1797281153 38
1797281158 21
1797281163 21
1797281168 21
1797281173 21
1797281178 21
1797281183 21
1797281188 22
1797281193 22
1797281198 22
1797281203 22
1797281208 25
```
</details>

---

