---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-22 07:08:56 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 44 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 75 |
| Sample Rate | 1.25/sec |
| Health Score | 78% |
| Threads | 10 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 11 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (2 unique values: 44-64 cores)</summary>

```
1797941057 44
1797941062 44
1797941067 64
1797941072 64
1797941077 64
1797941082 64
1797941087 64
1797941092 64
1797941097 64
1797941102 64
1797941107 64
1797941112 64
1797941117 64
1797941122 64
1797941127 64
1797941132 64
1797941137 64
1797941142 64
1797941147 64
1797941152 64
```
</details>

---

