---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 16:44:32 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 90 |
| Sample Rate | 1.50/sec |
| Health Score | 94% |
| Threads | 8 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 10 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797630082 30
1797630087 30
1797630092 30
1797630097 30
1797630102 30
1797630107 30
1797630112 30
1797630117 30
1797630122 30
1797630127 30
1797630132 30
1797630137 30
1797630142 30
1797630147 30
1797630152 30
1797630157 30
1797630162 30
1797630167 30
1797630172 30
1797630177 30
```
</details>

---

