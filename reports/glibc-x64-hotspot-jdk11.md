---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 15:49:22 EST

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
| CPU Cores (start) | 52 |
| CPU Cores (end) | 26 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 131 |
| Sample Rate | 2.18/sec |
| Health Score | 136% |
| Threads | 10 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 8 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 24-52 cores)</summary>

```
1797281105 52
1797281110 52
1797281115 52
1797281120 52
1797281125 52
1797281130 52
1797281135 24
1797281140 24
1797281145 24
1797281150 24
1797281155 24
1797281160 24
1797281165 24
1797281170 24
1797281175 24
1797281180 24
1797281185 24
1797281190 24
1797281195 24
1797281200 24
```
</details>

---

