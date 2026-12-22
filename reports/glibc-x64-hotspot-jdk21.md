---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 07:08:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 53 |
| CPU Cores (end) | 70 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 124 |
| Sample Rate | 2.07/sec |
| Health Score | 129% |
| Threads | 10 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 8 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (3 unique values: 53-70 cores)</summary>

```
1797941077 53
1797941082 53
1797941087 53
1797941092 53
1797941097 53
1797941102 53
1797941107 53
1797941112 62
1797941117 62
1797941122 53
1797941127 53
1797941132 53
1797941137 53
1797941142 53
1797941147 53
1797941152 53
1797941157 53
1797941162 70
1797941167 70
1797941172 70
```
</details>

---

