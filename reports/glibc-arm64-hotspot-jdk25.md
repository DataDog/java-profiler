---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-15 14:35:27 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 75 |
| Sample Rate | 1.25/sec |
| Health Score | 78% |
| Threads | 8 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 7 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 44-64 cores)</summary>

```
1797363119 46
1797363124 46
1797363129 46
1797363134 64
1797363139 64
1797363144 64
1797363149 44
1797363154 44
1797363159 44
1797363165 44
1797363170 44
1797363175 44
1797363180 44
1797363185 44
1797363190 44
1797363195 44
1797363200 44
1797363205 44
1797363210 44
1797363215 44
```
</details>

---

