---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-22 11:38:41 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 85 |
| CPU Cores (end) | 78 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 131 |
| Sample Rate | 2.18/sec |
| Health Score | 136% |
| Threads | 8 |
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 5 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (4 unique values: 78-96 cores)</summary>

```
1797957147 85
1797957152 85
1797957157 87
1797957162 87
1797957167 87
1797957172 87
1797957177 87
1797957182 87
1797957187 87
1797957192 87
1797957197 87
1797957202 87
1797957207 96
1797957212 96
1797957217 96
1797957222 96
1797957227 96
1797957232 96
1797957237 96
1797957242 87
```
</details>

---

