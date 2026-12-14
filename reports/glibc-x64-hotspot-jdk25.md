---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-14 15:49:22 EST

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
| CPU Cores (start) | 68 |
| CPU Cores (end) | 90 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 69 |
| Sample Rate | 1.15/sec |
| Health Score | 72% |
| Threads | 10 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 9 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (3 unique values: 68-90 cores)</summary>

```
1797281118 68
1797281123 68
1797281128 68
1797281133 70
1797281138 70
1797281143 70
1797281148 70
1797281153 68
1797281158 68
1797281163 68
1797281168 68
1797281173 90
1797281178 90
1797281183 90
1797281188 90
1797281193 90
1797281198 90
1797281203 90
1797281208 90
1797281213 90
```
</details>

---

